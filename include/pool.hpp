#pragma once
#include <condition_variable>
#include <functional>
#include <future>
#include <queue>
#include <thread>
#include <vector>

namespace ride {
class Pool {
    std::mutex mutex;
    std::condition_variable work, space;
    std::queue<std::function<void()>> queue;
    std::vector<std::thread> threads;
    size_t capacity;
    bool closed = false;
    void worker() {
        for (;;) {
            std::unique_lock lock(mutex);
            work.wait(lock, [&] { return closed || !queue.empty(); });
            if (queue.empty())
                return;
            auto task = std::move(queue.front());
            queue.pop();
            lock.unlock();
            space.notify_one();
            task();
        }
    }
    void stop() {
        {
            std::lock_guard lock(mutex);
            closed = true;
        }
        work.notify_all();
        space.notify_all();
        for (auto &t : threads)
            t.join();
    }

  public:
    explicit Pool(size_t count, size_t cap = 64) : capacity(cap) {
        if (!count || !cap)
            throw std::invalid_argument("zero pool size");
        threads.reserve(count);
        try {
            while (count--)
                threads.emplace_back([this] { worker(); });
        } catch (...) {
            stop();
            throw;
        }
    }
    ~Pool() { stop(); }
    template <class F> auto submit(F f) {
        auto task = std::make_shared<std::packaged_task<std::invoke_result_t<F>()>>(std::move(f));
        auto result = task->get_future();
        std::unique_lock lock(mutex);
        space.wait(lock, [&] { return closed || queue.size() < capacity; });
        if (closed)
            throw std::runtime_error("pool closed");
        queue.emplace([task] { (*task)(); });
        lock.unlock();
        work.notify_one();
        return result;
    }
};
} // namespace ride

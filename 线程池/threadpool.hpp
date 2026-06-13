#pragma once
#include <iostream>
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <future>

class ThreadPool {
public:
    // 构造函数：创建 numThreads 个工作线程
    ThreadPool(size_t numThreads) : stop(false) {
        for (size_t i = 0; i < numThreads; i++) {
            workers.emplace_back([this] {
                while (true) {
                    std::function<void()> task;
                    {
                        // 加锁等待任务
                        std::unique_lock<std::mutex> lock(queueMutex);
                        condition.wait(lock, [this] {
                            return stop || !taskQueue.empty();
                        });

                        if (stop && taskQueue.empty()) return;

                        // 取出任务
                        task = std::move(taskQueue.front());
                        taskQueue.pop();
                    }
                    // 执行任务
                    task();
                }
            });
        }
        std::cout << "[ThreadPool] Started with " << numThreads << " threads" << std::endl;
    }

    // 提交任务，返回 future 可获取结果
    template<typename F, typename... Args>
    auto submit(F&& f, Args&&... args) -> std::future<decltype(f(args...))> {
        using ReturnType = decltype(f(args...));

        auto task = std::make_shared<std::packaged_task<ReturnType()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );

        std::future<ReturnType> result = task->get_future();

        {
            std::lock_guard<std::mutex> lock(queueMutex);
            if (stop) throw std::runtime_error("ThreadPool is stopped");
            taskQueue.emplace([task]() { (*task)(); });
        }

        condition.notify_one();
        return result;
    }

    // 析构函数：等待所有线程完成
    ~ThreadPool() {
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            stop = true;
        }
        condition.notify_all();
        for (std::thread& worker : workers) {
            worker.join();
        }
        std::cout << "[ThreadPool] Shutdown complete" << std::endl;
    }

private:
    std::vector<std::thread> workers;       // 工作线程
    std::queue<std::function<void()>> taskQueue; // 任务队列
    std::mutex queueMutex;                  // 保护任务队列
    std::condition_variable condition;      // 通知工作线程
    bool stop;                              // 停止标志
};
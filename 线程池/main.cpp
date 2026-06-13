#include <iostream>
#include <chrono>
#include <vector>
#include "threadpool.hpp"

// 模拟一个耗时任务
int heavyTask(int id, int seconds) {
    std::cout << "[Task " << id << "] Started on thread " 
              << std::this_thread::get_id() << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(seconds));
    std::cout << "[Task " << id << "] Done" << std::endl;
    return id * 10;
}

int main() {
    std::cout << "=== Thread Pool Test ===" << std::endl;

    // 创建 4 个线程的线程池
    ThreadPool pool(4);

    // 提交 8 个任务
    std::vector<std::future<int>> results;
    for (int i = 1; i <= 8; i++) {
        results.emplace_back(pool.submit(heavyTask, i, 1));
    }

    // 获取所有结果
    std::cout << "\n=== Results ===" << std::endl;
    for (int i = 0; i < 8; i++) {
        std::cout << "Task " << i+1 << " result: " << results[i].get() << std::endl;
    }

    return 0;
}
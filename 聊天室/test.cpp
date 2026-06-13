#include <iostream>
#include <thread>
int main() {
    std::thread t([]{ std::cout << "线程运行成功！" << std::endl; });
    t.join();
    std::cout << "主线程完成" << std::endl;
    return 0;
}
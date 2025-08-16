#include <thread>
#include <chrono>
#include <iostream>

#include "threadpool.h"

int main() {
    unsigned n = std::thread::hardware_concurrency();
    if (n == 0) n = 1; // fallback

    ThreadPool pool(static_cast<int>(n));
    pool.start();

    for (int i = 0; i < 10; ++i) {
        int task_id = i;
        pool.enqueue([task_id]{
            // print atomically so lines don't interleave
            std::cout << "  task " << task_id << " says hi" << std::endl;

            // simulate work so you can see threads being reused
            std::this_thread::sleep_for(std::chrono::milliseconds(100 + 10*task_id));
        });
    }
    
}
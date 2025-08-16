#ifndef THREADPOOL_H
#define THREADPOOL_H


#include <mutex>
#include <queue>
#include <thread>
#include <vector>
#include <iostream>
#include <functional>
#include <condition_variable>

class ThreadPool {

private:
    std::mutex m;
    int m_workers;
    bool m_stopping = false;
    std::condition_variable cv;
    std::vector<std::thread> threads;
    std::queue<std::function<void()>> m_queue;
    
    std::mutex log_m;

    void workerThread() {
        for (;;) {
            std::function<void()> job;
            {
                std::unique_lock<std::mutex> lock(m);
                cv.wait(lock, [this]{ return m_stopping || !m_queue.empty();});

                if (m_stopping && m_queue.empty()) return;

                job = std::move(m_queue.front());
                m_queue.pop();
            }

            {   // Can Remove in Practice -> Just for Visualising!
                std::lock_guard<std::mutex> lg(log_m);
                std::cout << "[worker] thread " << std::this_thread::get_id()
                          << " running a job" << std::endl;
            }

            // Add try/catch block
            job();
        }
    }

public:
    explicit ThreadPool(int num): m_workers{num} {}

    //delete copy semantics
    ThreadPool(const ThreadPool& t) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;


    void start() {
        if (!threads.empty()) return;

        //reserve the m_workers
        threads.reserve(static_cast<size_t>(m_workers));
        for (int i=0; i<m_workers; i++) {
            threads.emplace_back(&ThreadPool::workerThread, this);
        }
    }

    void stop() {
        {
            std::lock_guard<std::mutex> lock(m);
            if (m_stopping) return; 
            m_stopping = true;
        }                      
        cv.notify_all();       // wake *all* waiting workers to re-check predicate
        for (auto& t : threads)
            if (t.joinable()) t.join();
    }
   

    //make it a template function in the future
    void enqueue(std::function<void()> f) {
        {
            std::lock_guard<std::mutex> lock(m);
            m_queue.push(f);
        }
        cv.notify_one();
        
    }

    ~ThreadPool() {
        stop();  // RAII
    }

};

#endif
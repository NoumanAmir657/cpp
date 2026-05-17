#include <iostream>
#include <mutex>
#include <thread>
#include <chrono>

class Counter {
    public:
        Counter() : value(0) {}
        void increment() {
            std::lock_guard<std::mutex> guard(lock);
            value++;
        }
        int getCount() const {
            std::lock_guard<std::mutex> guard(lock);
            return value;
        }
    private:
        int value;
        // This is marked mutable so that const methods can call lock/unlock
        // on it. lock/unlock change the state of mutex object so in order to
        // call them in a const method, the mutex must be mutable.
        mutable std::mutex lock;
};

int main() {
    Counter counter;
    const int increments = 2000000;

    auto start = std::chrono::steady_clock::now();

    std::thread t1([&]() {
        for (int i = 0; i < increments; ++i) {
            counter.increment();
        }
    });

    std::thread t2([&]() {
        for (int i = 0; i < increments; ++i) {
            counter.increment();
        }
    });

    t1.join();
    t2.join();

    auto end = std::chrono::steady_clock::now();


    std::chrono::duration<double, std::milli> duration = end - start;
    std::cout << "Time taken: " << duration.count() << " ms" << std::endl;
    std::cout << "Final Counter Value: " << counter.getCount() << std::endl;

    return 0;
}

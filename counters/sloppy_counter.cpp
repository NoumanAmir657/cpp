#include <iostream>
#include <mutex>
#include <thread>
#include <chrono>

#define THREADS 2

class SloppyCounter {
    public:
        SloppyCounter() {}

        void increment(int threadID) {
            std::lock_guard<std::mutex> guard(lLocks[threadID]);
            value[threadID].val++;
            if (value[threadID].val >= threshold) {
                std::lock_guard<std::mutex> gGuard(gLock);
                gValue += value[threadID].val;
                value[threadID].val = 0;
            }
        }

        int getSloppyCount() const {
            std::lock_guard<std::mutex> guard(gLock);
            return gValue;
        }

        int getExactCount() const {
            std::lock_guard<std::mutex> guard(gLock);
            int total = gValue;
            for(int i = 0; i < THREADS; ++i) {
                std::lock_guard<std::mutex> lGuard(lLocks[i]);
                total += value[i].val;
            }
            return total;
        }

    private:
        struct alignas(64) Value {
            int val = 0;
        };

        Value value[THREADS];
        int gValue = 0;

        mutable std::mutex gLock;
        mutable std::mutex lLocks[THREADS];
        int threshold = 100;
};

int main() {
    SloppyCounter counter;
    const int increments = 2000000;

    auto start = std::chrono::steady_clock::now();

    std::thread t1([&]() {
        for (int i = 0; i < increments; ++i) {
            counter.increment(0);
        }
    });

    std::thread t2([&]() {
        for (int i = 0; i < increments; ++i) {
            counter.increment(1);
        }
    });

    t1.join();
    t2.join();

    auto end = std::chrono::steady_clock::now();

    std::chrono::duration<double, std::milli> duration = end - start;
    std::cout << "Time taken: " << duration.count() << " ms" << std::endl;
    std::cout << "Sloppy Value: " << counter.getSloppyCount() << std::endl;
    std::cout << "Exact Value:  " << counter.getExactCount() << std::endl;

    return 0;
}

#include <iostream>
#include <atomic>
#include <thread>
#include <chrono>

#define THREADS 2

class SloppyCounter {
    public:
        SloppyCounter() : gValue(0) {}

        void increment(int threadID) {
            // fetch_add returns the value PRIOR to the addition.
            // We add 1 to the result to get the "current" local value.
            int currentLocal = value[threadID].val.fetch_add(1) + 1;

            if (currentLocal >= threshold) {
                // exchange(0) atomically swaps the value with 0 and
                // returns the amount that was actually there.
                int amountToTransfer = value[threadID].val.exchange(0);

                // Add the harvested amount to the global counter
                gValue.fetch_add(amountToTransfer);
            }
        }

        int getSloppyCount() const {
            return gValue.load();
        }

        int getExactCount() const {
            int total = gValue.load();

            for(int i = 0; i < THREADS; ++i) {
                total += value[i].val.load();
            }
            return total;
        }

    private:
        struct alignas(64) Value {
            std::atomic<int> val{0};
        };

        Value value[THREADS];
        std::atomic<int> gValue;
        int threshold = 100;
};

int main() {
    SloppyCounter counter;
    const int increments = 2000000;

    auto start = std::chrono::steady_clock::now();

    std::thread t1([&]() {
        for (int i = 0; i < increments; ++i) counter.increment(0);
    });

    std::thread t2([&]() {
        for (int i = 0; i < increments; ++i) counter.increment(1);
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

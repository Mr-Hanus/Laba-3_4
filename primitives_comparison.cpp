#include "race_tasks.h"
#include "prim_sync.h"
#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <string>
#include <mutex>

using namespace std;
using namespace std::chrono;

const int kNumThreads = 4;

template<typename WorkFunc, typename SyncType>
void run_benchmark(const string& benchmarkName, WorkFunc work, SyncType& sync) {
    cout << "Running: " << benchmarkName << " ... " << flush;

    string sharedTextBuffer;
    sharedTextBuffer.reserve(kNumThreads * kIterationsPerThread);

    auto tStart = high_resolution_clock::now();

    vector<thread> workerThreads;
    workerThreads.reserve(kNumThreads);
    for (int threadIndex = 0; threadIndex < kNumThreads; ++threadIndex) {
        workerThreads.emplace_back(work, ref(sharedTextBuffer), ref(sync));
    }

    for (auto& th : workerThreads) {
        th.join();
    }

    auto tEnd = high_resolution_clock::now();
    auto elapsedUs = duration_cast<microseconds>(tEnd - tStart).count();

    if (sharedTextBuffer.size() != (size_t)(kNumThreads * kIterationsPerThread)) {
        cout << "[SIZE ERROR] ";
    }

    cout << "Time: " << elapsedUs << " microseconds" << endl;
}

void runPrimitivesComparisonTask() {
    cout << "\n=== Task 1: Synchronization Primitives Comparison ===" << endl;
    cout << "Number of threads: " << kNumThreads
        << ", Iterations per thread: " << kIterationsPerThread << "\n\n";

    {
        std::mutex stdMutex;
        run_benchmark("std::mutex", race_with_mutex, stdMutex);
    }

    {
        SpinLock spinLock;
        run_benchmark("SpinLock", race_with_spinlock, spinLock);
    }

    {
        SpinWaitMutex spinWaitMutex;
        run_benchmark("SpinWaitMutex", race_with_spinwait_mutex, spinWaitMutex);
    }

    {
        Monitor monitor;
        run_benchmark("Monitor", race_with_monitor, monitor);
    }

    {
        CountingSemaphore semaphore(1);
        run_benchmark("CountingSemaphore", race_with_counting_semaphore, semaphore);
    }

    {
        // Барьер - особый случай
        cout << "\n--- Barrier Test ---" << endl;
        cout << "Note: Barrier synchronizes threads, doesn't protect shared data directly" << endl;

        Barrier barrier(kNumThreads);

        cout << "Running: Barrier ... " << flush;

        string sharedTextBuffer;
        sharedTextBuffer.reserve(kNumThreads * kIterationsPerThread);

        auto tStart = high_resolution_clock::now();

        vector<thread> workerThreads;
        workerThreads.reserve(kNumThreads);
        for (int threadIndex = 0; threadIndex < kNumThreads; ++threadIndex) {
            workerThreads.emplace_back(race_with_barrier,
                ref(sharedTextBuffer),
                ref(barrier));
        }

        for (auto& th : workerThreads) {
            th.join();
        }

        auto tEnd = high_resolution_clock::now();
        auto elapsedUs = duration_cast<microseconds>(tEnd - tStart).count();

        if (sharedTextBuffer.size() != (size_t)(kNumThreads * kIterationsPerThread)) {
            cout << "[SIZE ERROR] ";
        }

        cout << "Time: " << elapsedUs << " microseconds" << endl;
    }

    cout << "\nTask 1 completed!" << endl;
}
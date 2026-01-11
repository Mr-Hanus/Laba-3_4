#pragma once
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <random>
#include <atomic>
#include <chrono>
#include <memory>

class DiningPhilosophers {
public:
    DiningPhilosophers(int numPhilosophers = 5);
    ~DiningPhilosophers();

    void runSimulation(int simulationTimeSeconds = 30);
    void printStatistics() const;

private:
    struct Philosopher {
        int id;
        int mealsEaten = 0;
        int thinkingTime = 0;
        int eatingTime = 0;
        int waitingTime = 0;
        std::thread thread;

        Philosopher(int id) : id(id) {}
    };

    int numPhilosophers_;
    std::vector<Philosopher> philosophers_;
    std::vector<std::unique_ptr<std::mutex>> forks_;  // Изменили на умные указатели
    std::mutex tableMutex_;
    std::condition_variable tableCV_;
    std::atomic<bool> running_{ false };
    std::atomic<int> philosophersAtTable_{ 0 };
    const int maxPhilosophersAtTable_;

    void philosopherLife(int id);
    void think(int id);
    bool tryEat(int id);
    void eat(int id);

    // Вспомогательные функции
    std::mutex* leftFork(int id) const { return forks_[id].get(); }
    std::mutex* rightFork(int id) const { return forks_[(id + 1) % numPhilosophers_].get(); }

    std::mt19937& getRandomGenerator();
};
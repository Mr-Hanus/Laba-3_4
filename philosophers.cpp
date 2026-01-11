#include "philosophers.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>

DiningPhilosophers::DiningPhilosophers(int numPhilosophers)
    : numPhilosophers_(numPhilosophers)
    , maxPhilosophersAtTable_(numPhilosophers - 1)
{
    philosophers_.reserve(numPhilosophers_);
    for (int i = 0; i < numPhilosophers_; ++i) {
        philosophers_.emplace_back(i);
    }

    // Создаем мьютексы через unique_ptr
    forks_.reserve(numPhilosophers_);
    for (int i = 0; i < numPhilosophers_; ++i) {
        forks_.push_back(std::make_unique<std::mutex>());
    }
}

DiningPhilosophers::~DiningPhilosophers() {
    running_ = false;
    for (auto& philosopher : philosophers_) {
        if (philosopher.thread.joinable()) {
            philosopher.thread.join();
        }
    }
}

std::mt19937& DiningPhilosophers::getRandomGenerator() {
    static thread_local std::mt19937 generator(std::random_device{}());
    return generator;
}

void DiningPhilosophers::think(int id) {
    std::uniform_int_distribution<> thinkDist(100, 2000);
    int thinkTime = thinkDist(getRandomGenerator());

    auto start = std::chrono::steady_clock::now();

    {
        std::lock_guard<std::mutex> lock(tableMutex_);
        philosophers_[id].thinkingTime += thinkTime;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(thinkTime));
}

bool DiningPhilosophers::tryEat(int id) {
    // Проверяем, можно ли войти в столовую
    {
        std::unique_lock<std::mutex> lock(tableMutex_);
        tableCV_.wait(lock, [this]() {
            return philosophersAtTable_ < maxPhilosophersAtTable_;
            });

        philosophersAtTable_++;
    }

    // Стратегия для избежания deadlock: 
    // Четные философы берут сначала левую вилку, нечетные - правую
    std::mutex* firstFork = nullptr;
    std::mutex* secondFork = nullptr;

    if (id % 2 == 0) {
        // Четные: левая, затем правая
        firstFork = leftFork(id);
        secondFork = rightFork(id);
    }
    else {
        // Нечетные: правая, затем левая
        firstFork = rightFork(id);
        secondFork = leftFork(id);
    }

    // Пытаемся взять первую вилку
    std::unique_lock<std::mutex> firstLock(*firstFork, std::defer_lock);

    if (!firstLock.try_lock()) {
        // Не удалось взять первую вилку
        {
            std::lock_guard<std::mutex> lock(tableMutex_);
            philosophersAtTable_--;
        }
        tableCV_.notify_all();
        return false;
    }

    // Пытаемся взять вторую вилку
    std::unique_lock<std::mutex> secondLock(*secondFork, std::defer_lock);

    if (!secondLock.try_lock()) {
        // Не удалось взять вторую вилку - освобождаем первую
        firstLock.unlock();
        {
            std::lock_guard<std::mutex> lock(tableMutex_);
            philosophersAtTable_--;
        }
        tableCV_.notify_all();
        return false;
    }

    // Успешно взяли обе вилки
    return true;
}

void DiningPhilosophers::eat(int id) {
    std::uniform_int_distribution<> eatDist(100, 1500);
    int eatTime = eatDist(getRandomGenerator());

    auto start = std::chrono::steady_clock::now();

    {
        std::lock_guard<std::mutex> lock(tableMutex_);
        philosophers_[id].eatingTime += eatTime;
        philosophers_[id].mealsEaten++;
    }

    // Эмулируем процесс еды
    std::this_thread::sleep_for(std::chrono::milliseconds(eatTime));

    // Вилки автоматически освобождаются при выходе из функции

    // Освобождаем место за столом
    {
        std::lock_guard<std::mutex> lock(tableMutex_);
        philosophersAtTable_--;
    }
    tableCV_.notify_all();
}

void DiningPhilosophers::philosopherLife(int id) {
    auto& philosopher = philosophers_[id];
    auto lastMealTime = std::chrono::steady_clock::now();

    while (running_) {
        // 1. Размышляем
        think(id);

        // 2. Пытаемся поесть
        auto waitStart = std::chrono::steady_clock::now();
        bool canEat = tryEat(id);
        auto waitEnd = std::chrono::steady_clock::now();

        if (!canEat) {
            // Не удалось получить вилки
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        // 3. Едим (вилки автоматически удерживаются до конца функции)
        eat(id);
        lastMealTime = std::chrono::steady_clock::now();

        // Обновляем время ожидания
        auto waitDuration = std::chrono::duration_cast<std::chrono::milliseconds>(
            waitEnd - waitStart).count();
        philosopher.waitingTime += static_cast<int>(waitDuration);

        // Проверяем голод
        auto now = std::chrono::steady_clock::now();
        auto timeSinceLastMeal = std::chrono::duration_cast<std::chrono::seconds>(
            now - lastMealTime).count();

        if (timeSinceLastMeal > 10) {
            std::lock_guard<std::mutex> lock(tableMutex_);
            std::cout << "Philosopher " << id << " is STARVING! ("
                << timeSinceLastMeal << " seconds since last meal)" << std::endl;
        }
    }
}

void DiningPhilosophers::runSimulation(int simulationTimeSeconds) {
    std::cout << "\n=== Dining Philosophers Simulation ===" << std::endl;
    std::cout << "Number of philosophers: " << numPhilosophers_ << std::endl;
    std::cout << "Simulation time: " << simulationTimeSeconds << " seconds" << std::endl;
    std::cout << "Max philosophers at table: " << maxPhilosophersAtTable_
        << " (to prevent deadlock)" << std::endl;
    std::cout << "\nStarting simulation..." << std::endl;

    running_ = true;

    // Запускаем потоки философов
    for (int i = 0; i < numPhilosophers_; ++i) {
        philosophers_[i].thread = std::thread(
            &DiningPhilosophers::philosopherLife, this, i);
    }

    // Запускаем таймер симуляции
    auto startTime = std::chrono::steady_clock::now();

    // Периодически выводим статистику
    while (true) {
        auto currentTime = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            currentTime - startTime).count();

        if (elapsed >= simulationTimeSeconds) {
            break;
        }

        if (elapsed % 5 == 0) {  // Каждые 5 секунд
            std::lock_guard<std::mutex> lock(tableMutex_);
            std::cout << "\n[Time: " << elapsed << "s] ";
            std::cout << "Philosophers at table: " << philosophersAtTable_
                << "/" << maxPhilosophersAtTable_ << std::endl;

            // Выводим краткую статистику
            for (int i = 0; i < std::min(3, numPhilosophers_); ++i) {
                std::cout << "  P" << i << ": " << philosophers_[i].mealsEaten
                    << " meals" << std::endl;
            }
            if (numPhilosophers_ > 3) {
                std::cout << "  ..." << std::endl;
            }
        }

        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    // Останавливаем симуляцию
    running_ = false;

    // Ждем завершения потоков
    for (auto& philosopher : philosophers_) {
        if (philosopher.thread.joinable()) {
            philosopher.thread.join();
        }
    }

    std::cout << "\nSimulation completed!" << std::endl;
}

void DiningPhilosophers::printStatistics() const {
    std::cout << "\n=== Final Statistics ===" << std::endl;
    std::cout << std::left << std::setw(5) << "ID"
        << std::setw(10) << "Meals"
        << std::setw(15) << "Thinking (ms)"
        << std::setw(15) << "Eating (ms)"
        << std::setw(15) << "Waiting (ms)"
        << std::setw(15) << "Meals/min" << std::endl;
    std::cout << std::string(75, '-') << std::endl;

    int totalMeals = 0;
    int totalThinking = 0;
    int totalEating = 0;
    int totalWaiting = 0;

    for (const auto& philosopher : philosophers_) {
        int mealsPerMinute = philosopher.mealsEaten * 60 / 30;  // За 30 секунд симуляции

        std::cout << std::left << std::setw(5) << philosopher.id
            << std::setw(10) << philosopher.mealsEaten
            << std::setw(15) << philosopher.thinkingTime
            << std::setw(15) << philosopher.eatingTime
            << std::setw(15) << philosopher.waitingTime
            << std::setw(15) << mealsPerMinute << std::endl;

        totalMeals += philosopher.mealsEaten;
        totalThinking += philosopher.thinkingTime;
        totalEating += philosopher.eatingTime;
        totalWaiting += philosopher.waitingTime;
    }

    std::cout << std::string(75, '-') << std::endl;
    std::cout << std::left << std::setw(5) << "Total"
        << std::setw(10) << totalMeals
        << std::setw(15) << totalThinking
        << std::setw(15) << totalEating
        << std::setw(15) << totalWaiting
        << std::setw(15) << "" << std::endl;

    std::cout << "\n=== Analysis ===" << std::endl;
    std::cout << "Average meals per philosopher: "
        << static_cast<double>(totalMeals) / numPhilosophers_ << std::endl;
    std::cout << "Total simulation time: 30 seconds" << std::endl;
    std::cout << "Efficiency (eating/thinking ratio): "
        << static_cast<double>(totalEating) / totalThinking * 100 << "%" << std::endl;

    // Проверка на голод
    bool starvationDetected = false;
    for (const auto& philosopher : philosophers_) {
        if (philosopher.mealsEaten == 0) {
            std::cout << "\n WARNING: Philosopher " << philosopher.id
                << " STARVED (0 meals)" << std::endl;
            starvationDetected = true;
        }
        else if (philosopher.mealsEaten < 2) {
            std::cout << "\n WARNING: Philosopher " << philosopher.id
                << " ate only " << philosopher.mealsEaten << " meals" << std::endl;
            starvationDetected = true;
        }
    }

    if (!starvationDetected) {
        std::cout << "\n No starvation detected! All philosophers ate enough." << std::endl;
    }

    // Проверка на deadlock
    if (totalMeals > 0) {
        std::cout << " No deadlock detected! Philosophers are eating." << std::endl;
    }
    else {
        std::cout << "\n DEADLOCK DETECTED! No meals were eaten." << std::endl;
    }
}
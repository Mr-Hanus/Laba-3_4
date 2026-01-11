#include "task_selector.h"
#include "date_checker.h"
#include "primitives_comparison.h"
#include "philosophers.h"
#include <iostream>
#include <limits>

void TaskSelector::showMenu() {
    std::cout << "========================================" << std::endl;
    std::cout << "         LABORATORY WORK #4" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Select task to run:" << std::endl;
    std::cout << "1. Synchronization primitives comparison" << std::endl;
    std::cout << "2. Date validation (multithreaded)" << std::endl;
    std::cout << "3. Dining philosophers problem" << std::endl;
    std::cout << "0. Exit" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Your choice: ";
}

TaskSelector::Task TaskSelector::getSelectedTask() {
    int choice;
    std::cin >> choice;

    switch (choice) {
    case 1: return Task::PRIMITIVES_COMPARISON;
    case 2: return Task::DATE_VALIDATION;
    case 3: return Task::DINING_PHILOSOPHERS;
    case 0: return Task::NONE;
    default:
        std::cout << "Invalid choice. Please try again." << std::endl;
        return Task::NONE;
    }
}

void TaskSelector::executeTask(Task task) {
    switch (task) {
    case Task::PRIMITIVES_COMPARISON:
        runPrimitivesComparison();
        break;
    case Task::DATE_VALIDATION:
        runDateValidation();
        break;
    case Task::DINING_PHILOSOPHERS:
        runDiningPhilosophers();
        break;
    case Task::NONE:
        std::cout << "Exiting program." << std::endl;
        break;
    }
}

void TaskSelector::runPrimitivesComparison() {
    runPrimitivesComparisonTask();
}

void TaskSelector::runDateValidation() {
    std::cout << "\n=== Task 2: Date Validation ===" << std::endl;

    int totalDates, numThreads;

    std::cout << "Enter number of dates to check (recommended 100000-1000000): ";
    std::cin >> totalDates;

    std::cout << "Enter number of threads (recommended 4-8): ";
    std::cin >> numThreads;

    if (totalDates <= 0 || numThreads <= 0) {
        std::cout << "Error: values must be positive!" << std::endl;
        return;
    }

    DateChecker::runPerformanceTest(totalDates, numThreads);
}

void TaskSelector::runDiningPhilosophers() {
    std::cout << "\n=== Task 3: Dining Philosophers Problem ===" << std::endl;

    int numPhilosophers;
    int simulationTime;

    std::cout << "Enter number of philosophers (5-20, default 5): ";
    std::cin >> numPhilosophers;

    if (numPhilosophers < 2 || numPhilosophers > 20) {
        std::cout << "Invalid number. Using default: 5" << std::endl;
        numPhilosophers = 5;
    }

    std::cout << "Enter simulation time in seconds (10-60, default 30): ";
    std::cin >> simulationTime;

    if (simulationTime < 10 || simulationTime > 60) {
        std::cout << "Invalid time. Using default: 30" << std::endl;
        simulationTime = 30;
    }

    DiningPhilosophers philosophers(numPhilosophers);
    philosophers.runSimulation(simulationTime);
    philosophers.printStatistics();
}
#include "date_checker.h"
#include <iostream>
#include <random>
#include <thread>
#include <mutex>
#include <algorithm>
#include <iomanip>
#include <sstream>

std::vector<Date> DateChecker::generateDates(int count) {
    std::vector<Date> dates;
    dates.reserve(count);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dayDist(1, 35);
    std::uniform_int_distribution<> monthDist(1, 15);
    std::uniform_int_distribution<> yearDist(1900, 2100);

    for (int i = 0; i < count; ++i) {
        dates.emplace_back(dayDist(gen), monthDist(gen), yearDist(gen));
    }

    return dates;
}

bool DateChecker::isValidDate(int day, int month, int year) {
    if (year < 1 || month < 1 || month > 12 || day < 1) {
        return false;
    }

    static const int daysInMonth[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    bool isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);

    int maxDays = daysInMonth[month - 1];
    if (month == 2 && isLeap) {
        maxDays = 29;
    }

    return day <= maxDays;
}

bool DateChecker::isValidDate(const Date& date) {
    return isValidDate(date.day, date.month, date.year);
}

std::vector<Date> DateChecker::checkDatesSequential(const std::vector<Date>& dates) {
    std::vector<Date> invalidDates;

    auto start = std::chrono::high_resolution_clock::now();

    for (const auto& date : dates) {
        if (!isValidDate(date)) {
            invalidDates.push_back(date);
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

    std::cout << "Sequential check: " << duration.count() << " microseconds" << std::endl;

    return invalidDates;
}

std::vector<Date> DateChecker::checkDatesParallel(const std::vector<Date>& dates, int numThreads) {
    std::vector<Date> invalidDates;
    std::mutex resultMutex;

    auto start = std::chrono::high_resolution_clock::now();

    size_t chunkSize = dates.size() / numThreads;
    std::vector<std::thread> threads;

    for (int i = 0; i < numThreads; ++i) {
        size_t startIdx = i * chunkSize;
        size_t endIdx = (i == numThreads - 1) ? dates.size() : startIdx + chunkSize;

        threads.emplace_back([&dates, &invalidDates, &resultMutex, startIdx, endIdx]() {
            std::vector<Date> localInvalid;

            for (size_t j = startIdx; j < endIdx; ++j) {
                if (!isValidDate(dates[j])) {
                    localInvalid.push_back(dates[j]);
                }
            }

            std::lock_guard<std::mutex> lock(resultMutex);
            invalidDates.insert(invalidDates.end(), localInvalid.begin(), localInvalid.end());
            });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

    std::cout << "Parallel check (" << numThreads << " threads): "
        << duration.count() << " microseconds" << std::endl;

    return invalidDates;
}

std::string DateChecker::formatDate(const Date& date) {
    std::stringstream ss;
    ss << std::setw(2) << std::setfill('0') << date.day << "."
        << std::setw(2) << std::setfill('0') << date.month << "."
        << std::setw(4) << date.year;
    return ss.str();
}

void DateChecker::runPerformanceTest(int totalDates, int numThreads) {
    std::cout << "\n=== Date Validation Performance Test ===" << std::endl;
    std::cout << "Total dates: " << totalDates << std::endl;
    std::cout << "Number of threads: " << numThreads << std::endl;

    std::cout << "\nGenerating " << totalDates << " random dates..." << std::endl;
    auto dates = generateDates(totalDates);

    std::cout << "\n--- Sequential Check ---" << std::endl;
    auto invalidSeq = checkDatesSequential(dates);

    std::cout << "\n--- Parallel Check ---" << std::endl;
    auto invalidPar = checkDatesParallel(dates, numThreads);

    std::cout << "\n=== Results ===" << std::endl;
    std::cout << "Total dates: " << totalDates << std::endl;
    std::cout << "Invalid dates found: " << std::endl;
    std::cout << "  - Sequential: " << invalidSeq.size() << std::endl;
    std::cout << "  - Parallel: " << invalidPar.size() << std::endl;

    if (!invalidPar.empty()) {
        std::cout << "\nFirst 10 invalid dates:" << std::endl;
        int count = 0;
        for (const auto& date : invalidPar) {
            if (count++ >= 10) break;
            std::cout << "  " << formatDate(date) << std::endl;
        }
        if (invalidPar.size() > 10) {
            std::cout << "  ... and " << (invalidPar.size() - 10) << " more" << std::endl;
        }
    }

    std::sort(invalidSeq.begin(), invalidSeq.end());
    std::sort(invalidPar.begin(), invalidPar.end());

    if (invalidSeq == invalidPar) {
        std::cout << "\n Sequential and parallel results match!" << std::endl;
    }
    else {
        std::cout << "\n Error: Results don't match!" << std::endl;
    }
}
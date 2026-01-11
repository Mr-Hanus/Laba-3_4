#pragma once
#include <vector>
#include <string>
#include <chrono>

struct Date {
    int day;
    int month;
    int year;

    Date(int d, int m, int y) : day(d), month(m), year(y) {}

    // Для сравнения дат при сортировке
    bool operator<(const Date& other) const {
        if (year != other.year) return year < other.year;
        if (month != other.month) return month < other.month;
        return day < other.day;
    }

    bool operator==(const Date& other) const {
        return day == other.day && month == other.month && year == other.year;
    }
};

class DateChecker {
public:
    static std::vector<Date> generateDates(int count);

    static bool isValidDate(const Date& date);
    static bool isValidDate(int day, int month, int year);

    static std::vector<Date> checkDatesSequential(const std::vector<Date>& dates);
    static std::vector<Date> checkDatesParallel(const std::vector<Date>& dates, int numThreads);

    static std::string formatDate(const Date& date);
    static void runPerformanceTest(int totalDates, int numThreads);
};
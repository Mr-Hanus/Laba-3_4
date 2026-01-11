#include <iostream>
#include "task_selector.h"

int main() {
    bool running = true;

    while (running) {
#ifdef _WIN32
        system("cls");

#else
        system("clear");
#endif

        TaskSelector::showMenu();
        auto task = TaskSelector::getSelectedTask();

        if (task == TaskSelector::Task::NONE) {
            running = false;
        }
        else {
#ifdef _WIN32
            system("cls");
#else
            system("clear");
#endif

            TaskSelector::executeTask(task);

            if (task != TaskSelector::Task::NONE) {
                std::cout << "\nPress Enter to return to menu...";
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cin.get();
            }
        }
    }

    return 0;
}
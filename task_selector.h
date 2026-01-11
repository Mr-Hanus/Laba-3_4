#pragma once

class TaskSelector {
public:
    enum class Task {
        NONE,
        PRIMITIVES_COMPARISON,
        DATE_VALIDATION,
        DINING_PHILOSOPHERS
    };

    static void showMenu();
    static Task getSelectedTask();
    static void executeTask(Task task);

private:
    static void runPrimitivesComparison();
    static void runDateValidation();
    static void runDiningPhilosophers();
};
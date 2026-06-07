#include <iostream>
#include <string>
#include <stdexcept>
#include <fstream>
#include <memory>
#include <ctime>
#include <vector>
#include <functional>

// Собственный класс исключения
class CorporateMealError : public std::exception {
private:
    std::string message;
    std::string errorCode;
    time_t timestamp;
    std::string formattedTime;

    std::string getFormattedTime() const {
        char buffer[26];
#ifdef _WIN32
        ctime_s(buffer, sizeof(buffer), &timestamp);
#else
        ctime_r(&timestamp, buffer);
#endif
        std::string result(buffer);
        // Удаляем символ новой строки
        if (!result.empty() && result.back() == '\n') {
            result.pop_back();
        }
        return result;
    }

public:
    CorporateMealError(const std::string& msg, const std::string& code = "UNKNOWN_ERROR")
        : message(msg), errorCode(code) {
        timestamp = std::time(nullptr);
        formattedTime = getFormattedTime();
    }

    const char* what() const noexcept override {
        static std::string fullMessage;
        fullMessage = "[" + errorCode + "] " + message +
            " (время: " + formattedTime + ")";
        return fullMessage.c_str();
    }

    std::string getErrorCode() const { return errorCode; }
    time_t getTimestamp() const { return timestamp; }
};

class SubsidyOutOfRangeError : public CorporateMealError {
public:
    SubsidyOutOfRangeError(double value)
        : CorporateMealError(
            "Сумма субсидии " + std::to_string(value) +
            " выходит за допустимый диапазон [0, 1000]",
            "SUBSIDY_OUT_OF_RANGE"
        ) {
    }
};

class EmployeeCountOutOfRangeError : public CorporateMealError {
public:
    EmployeeCountOutOfRangeError(int value)
        : CorporateMealError(
            "Количество сотрудников " + std::to_string(value) +
            " выходит за допустимый диапазон [1, 10000]",
            "EMPLOYEE_COUNT_OUT_OF_RANGE"
        ) {
    }
};

// Класс для демонстрации работы с ресурсами и блоком finally
class ResourceManager {
private:
    std::ofstream logFile;
    bool resourceAcquired;

public:
    ResourceManager() : resourceAcquired(false) {}

    void acquireResource() {
        logFile.open("corporate_meal.log", std::ios::app);
        if (logFile.is_open()) {
            resourceAcquired = true;
            std::cout << "Resource (log file) successfully opened" << std::endl;
        }
        else {
            throw std::runtime_error("Failed to open log file");
        }
    }

    void releaseResource() {
        if (resourceAcquired && logFile.is_open()) {
            logFile.close();
            std::cout << "Resource (log file) closed" << std::endl;
            resourceAcquired = false;
        }
    }

    void writeLog(const std::string& message) {
        if (resourceAcquired && logFile.is_open()) {
            // Получаем текущее время для лога
            time_t now = std::time(nullptr);
            char timeBuffer[26];
#ifdef _WIN32
            ctime_s(timeBuffer, sizeof(timeBuffer), &now);
#else
            ctime_r(&now, timeBuffer);
#endif
            std::string timeStr(timeBuffer);
            if (!timeStr.empty() && timeStr.back() == '\n') {
                timeStr.pop_back();
            }
            logFile << "[" << timeStr << "] " << message << std::endl;
        }
    }

    bool isResourceAcquired() const { return resourceAcquired; }
};

// Класс для эмуляции finally (RAII)
class FinallyGuard {
private:
    std::function<void()> cleanupFunction;
    bool released;

public:
    FinallyGuard(std::function<void()> cleanup)
        : cleanupFunction(cleanup), released(false) {
    }

    ~FinallyGuard() {
        if (!released && cleanupFunction) {
            cleanupFunction();
        }
    }

    void release() {
        released = true;
    }
};

// Функции валидации
void validateSubsidy(double subsidy) {
    if (subsidy < 0 || subsidy > 1000) {
        throw SubsidyOutOfRangeError(subsidy);
    }
}

void validateEmployeeCount(int count) {
    if (count < 1 || count > 10000) {
        throw EmployeeCountOutOfRangeError(count);
    }
}

void validateCorporateMealData(double subsidy, int employeeCount) {
    validateSubsidy(subsidy);
    validateEmployeeCount(employeeCount);
}

// Класс для управления корпоративным питанием
class CorporateMealProgram {
private:
    double subsidy;
    int employeeCount;

public:
    CorporateMealProgram(double sub, int count) : subsidy(sub), employeeCount(count) {
        validateCorporateMealData(sub, count);
    }

    double calculateTotalBudget() const {
        return subsidy * employeeCount;
    }

    void displayInfo() const {
        std::cout << "\n=== Corporate Meal Program Information ===" << std::endl;
        std::cout << "Subsidy per employee: " << subsidy << " rub." << std::endl;
        std::cout << "Number of employees: " << employeeCount << std::endl;
        std::cout << "Total budget: " << calculateTotalBudget() << " rub." << std::endl;
    }
};

// Демонстрация использования блока finally через RAII
void processCorporateMealData(double subsidy, int employeeCount) {
    ResourceManager resourceManager;
    FinallyGuard finallyGuard([&]() {
        std::cout << "\n[FINALLY] Releasing resources..." << std::endl;
        resourceManager.releaseResource();
        });

    try {
        std::cout << "\n--- Processing Corporate Meal Data ---" << std::endl;
        std::cout << "Validation attempt: subsidy=" << subsidy
            << ", employees=" << employeeCount << std::endl;

        resourceManager.acquireResource();

        validateCorporateMealData(subsidy, employeeCount);
        resourceManager.writeLog("Data validation passed: subsidy=" +
            std::to_string(subsidy) +
            ", employees=" + std::to_string(employeeCount));

        CorporateMealProgram program(subsidy, employeeCount);
        program.displayInfo();

        resourceManager.writeLog("Program created successfully. Budget=" +
            std::to_string(program.calculateTotalBudget()));

        std::cout << "\nData processed successfully!" << std::endl;

    }
    catch (const CorporateMealError& e) {
        std::cout << "\nCorporate Meal Error: " << e.what() << std::endl;
        if (resourceManager.isResourceAcquired()) {
            resourceManager.writeLog("Error: " + std::string(e.what()));
        }
        throw;

    }
    catch (const std::exception& e) {
        std::cout << "\nSystem error: " << e.what() << std::endl;
        if (resourceManager.isResourceAcquired()) {
            resourceManager.writeLog("System error: " + std::string(e.what()));
        }
        throw;
    }
}

// Функция для демонстрации всех сценариев
void demonstrateScenarios() {
    struct TestCase {
        double subsidy;
        int employeeCount;
        std::string description;
    };

    std::vector<TestCase> testCases = {
        {500.0, 100, "Valid data"},
        {1500.0, 100, "Subsidy too high (should cause error)"},
        {500.0, 15000, "Too many employees (should cause error)"},
        {-50.0, 100, "Negative subsidy (should cause error)"},
        {500.0, 0, "Zero employees (should cause error)"}
    };

    for (const auto& testCase : testCases) {
        std::cout << "\n========================================" << std::endl;
        std::cout << "Test: " << testCase.description << std::endl;
        std::cout << "========================================" << std::endl;

        try {
            processCorporateMealData(testCase.subsidy, testCase.employeeCount);
        }
        catch (const CorporateMealError& e) {
            std::cout << "Exception caught in main: " << e.what() << std::endl;
        }
        catch (const std::exception& e) {
            std::cout << "Standard exception caught: " << e.what() << std::endl;
        }

        std::cout << "\nMoving to next test case..." << std::endl;
    }
}

int main() {
    std::cout << "Corporate Meal System with Exception Handling" << std::endl;
    std::cout << "=============================================" << std::endl;

    demonstrateScenarios();

    std::cout << "\nAll tests completed." << std::endl;
    return 0;
}